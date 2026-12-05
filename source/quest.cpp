#include "bsdata.h"
#include "quest.h"

BSDATAC(job, 200)

job* last_job;

void create_job(questn type) {
	last_job = bsdata<job>::addz();
	if(!last_job)
		return;
	last_job->type = type;
}